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

bool CControllerConfigManager::GetIsKeyboardKeyDown(RsKeyCodes keycode)
{
	if (keycode < 255)
	{
		if (CPad::GetPad(PAD1)->GetChar(keycode))
			return true;
	}

	for (int32 i = 0; i < 12; i++)
	{
		if (i + rsF1 == keycode)
		{
			if (CPad::GetPad(PAD1)->GetF(i))
				return true;
		}
	}

	switch (keycode)
	{
	case rsESC:
		return CPad::GetPad(PAD1)->GetEscape();
	case rsINS:
		return CPad::GetPad(PAD1)->GetInsert();
	case rsDEL:
		return CPad::GetPad(PAD1)->GetDelete();
	case rsHOME:
		return CPad::GetPad(PAD1)->GetHome();
	case rsEND:
		return CPad::GetPad(PAD1)->GetEnd();
	case rsPGUP:
		return CPad::GetPad(PAD1)->GetPageUp();
	case rsPGDN:
		return CPad::GetPad(PAD1)->GetPageDown();
	case rsUP:
		return CPad::GetPad(PAD1)->GetUp();
	case rsDOWN:
		return CPad::GetPad(PAD1)->GetDown();
	case rsLEFT:
		return CPad::GetPad(PAD1)->GetLeft();
	case rsRIGHT:
		return CPad::GetPad(PAD1)->GetRight();
	case rsSCROLL:
		return CPad::GetPad(PAD1)->GetScrollLock();
	case rsPAUSE:
		return CPad::GetPad(PAD1)->GetPause();
	case rsNUMLOCK:
		return CPad::GetPad(PAD1)->GetNumLock();
	case rsDIVIDE:
		return CPad::GetPad(PAD1)->GetDivide();
	case rsTIMES:
		return CPad::GetPad(PAD1)->GetTimes();
	case rsMINUS:
		return CPad::GetPad(PAD1)->GetMinus();
	case rsPLUS:
		return CPad::GetPad(PAD1)->GetPlus();
	case rsPADENTER:
		return CPad::GetPad(PAD1)->GetPadEnter();
	case rsPADDEL:
		return CPad::GetPad(PAD1)->GetPadDel();
	case rsPADEND:
		return CPad::GetPad(PAD1)->GetPad1();
	case rsPADDOWN:
		return CPad::GetPad(PAD1)->GetPad2();
	case rsPADPGDN:
		return CPad::GetPad(PAD1)->GetPad3();
	case rsPADLEFT:
		return CPad::GetPad(PAD1)->GetPad4();
	case rsPAD5:
		return CPad::GetPad(PAD1)->GetPad5();
	case rsPADRIGHT:
		return CPad::GetPad(PAD1)->GetPad6();
	case rsPADHOME:
		return CPad::GetPad(PAD1)->GetPad7();
	case rsPADUP:
		return CPad::GetPad(PAD1)->GetPad8();
	case rsPADPGUP:
		return CPad::GetPad(PAD1)->GetPad9();
	case rsPADINS:
		return CPad::GetPad(PAD1)->GetPad0();
	case rsBACKSP:
		return CPad::GetPad(PAD1)->GetBackspace();
	case rsTAB:
		return CPad::GetPad(PAD1)->GetTab();
	case rsCAPSLK:
		return CPad::GetPad(PAD1)->GetCapsLock();
	case rsENTER:
		return CPad::GetPad(PAD1)->GetEnter();
	case rsLSHIFT:
		return CPad::GetPad(PAD1)->GetLeftShift();
	case rsSHIFT:
		return CPad::GetPad(PAD1)->GetShift();
	case rsRSHIFT:
		return CPad::GetPad(PAD1)->GetRightShift();
	case rsLCTRL:
		return CPad::GetPad(PAD1)->GetLeftCtrl();
	case rsRCTRL:
		return CPad::GetPad(PAD1)->GetRightCtrl();
	case rsLALT:
		return CPad::GetPad(PAD1)->GetLeftAlt();
	case rsRALT:
		return CPad::GetPad(PAD1)->GetRightAlt();
	case rsLWIN:
		return CPad::GetPad(PAD1)->GetLeftWin();
	case rsRWIN:
		return CPad::GetPad(PAD1)->GetRightWin();
	case rsAPPS:
		return CPad::GetPad(PAD1)->GetApps();
	default: break;
	}

	return false;
}

bool CControllerConfigManager::GetIsKeyboardKeyJustDown(RsKeyCodes keycode)
{
	if (keycode < 255)
	{
		if (CPad::GetPad(PAD1)->GetCharJustDown(keycode))
			return true;
	}

	for (int32 i = 0; i < 12; i++)
	{
		if (i + rsF1 == keycode)
		{
			if (CPad::GetPad(PAD1)->GetFJustDown(i))
				return true;
		}
	}

	switch (keycode)
	{
	case rsESC:
		return CPad::GetPad(PAD1)->GetEscapeJustDown();
	case rsINS:
		return CPad::GetPad(PAD1)->GetInsertJustDown();
	case rsDEL:
		return CPad::GetPad(PAD1)->GetDeleteJustDown();
	case rsHOME:
		return CPad::GetPad(PAD1)->GetHomeJustDown();
	case rsEND:
		return CPad::GetPad(PAD1)->GetEndJustDown();
	case rsPGUP:
		return CPad::GetPad(PAD1)->GetPageUpJustDown();
	case rsPGDN:
		return CPad::GetPad(PAD1)->GetPageDownJustDown();
	case rsUP:
		return CPad::GetPad(PAD1)->GetUpJustDown();
	case rsDOWN:
		return CPad::GetPad(PAD1)->GetDownJustDown();
	case rsLEFT:
		return CPad::GetPad(PAD1)->GetLeftJustDown();
	case rsRIGHT:
		return CPad::GetPad(PAD1)->GetRightJustDown();
	case rsSCROLL:
		return CPad::GetPad(PAD1)->GetScrollLockJustDown();
	case rsPAUSE:
		return CPad::GetPad(PAD1)->GetPauseJustDown();
	case rsNUMLOCK:
		return CPad::GetPad(PAD1)->GetNumLockJustDown();
	case rsDIVIDE:
		return CPad::GetPad(PAD1)->GetDivideJustDown();
	case rsTIMES:
		return CPad::GetPad(PAD1)->GetTimesJustDown();
	case rsMINUS:
		return CPad::GetPad(PAD1)->GetMinusJustDown();
	case rsPLUS:
		return CPad::GetPad(PAD1)->GetPlusJustDown();
	case rsPADENTER:
		return CPad::GetPad(PAD1)->GetPadEnterJustDown();
	case rsPADDEL:
		return CPad::GetPad(PAD1)->GetPadDelJustDown();
	case rsPADEND:
		return CPad::GetPad(PAD1)->GetPad1JustDown();
	case rsPADDOWN:
		return CPad::GetPad(PAD1)->GetPad2JustDown();
	case rsPADPGDN:
		return CPad::GetPad(PAD1)->GetPad3JustDown();
	case rsPADLEFT:
		return CPad::GetPad(PAD1)->GetPad4JustDown();
	case rsPAD5:
		return CPad::GetPad(PAD1)->GetPad5JustDown();
	case rsPADRIGHT:
		return CPad::GetPad(PAD1)->GetPad6JustDown();
	case rsPADHOME:
		return CPad::GetPad(PAD1)->GetPad7JustDown();
	case rsPADUP:
		return CPad::GetPad(PAD1)->GetPad8JustDown();
	case rsPADPGUP:
		return CPad::GetPad(PAD1)->GetPad9JustDown();
	case rsPADINS:
		return CPad::GetPad(PAD1)->GetPad0JustDown();
	case rsBACKSP:
		return CPad::GetPad(PAD1)->GetBackspaceJustDown();
	case rsTAB:
		return CPad::GetPad(PAD1)->GetTabJustDown();
	case rsCAPSLK:
		return CPad::GetPad(PAD1)->GetCapsLockJustDown();
	case rsENTER:
		return CPad::GetPad(PAD1)->GetReturnJustDown();
	case rsLSHIFT:
		return CPad::GetPad(PAD1)->GetLeftShiftJustDown();
	case rsSHIFT:
		return CPad::GetPad(PAD1)->GetShiftJustDown();
	case rsRSHIFT:
		return CPad::GetPad(PAD1)->GetRightShiftJustDown();
	case rsLCTRL:
		return CPad::GetPad(PAD1)->GetLeftCtrlJustDown();
	case rsRCTRL:
		return CPad::GetPad(PAD1)->GetRightCtrlJustDown();
	case rsLALT:
		return CPad::GetPad(PAD1)->GetLeftAltJustDown();
	case rsRALT:
		return CPad::GetPad(PAD1)->GetRightAltJustDown();
	case rsLWIN:
		return CPad::GetPad(PAD1)->GetLeftWinJustDown();
	case rsRWIN:
		return CPad::GetPad(PAD1)->GetRightWinJustDown();
	case rsAPPS:
		return CPad::GetPad(PAD1)->GetAppsJustDown();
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

#endif
