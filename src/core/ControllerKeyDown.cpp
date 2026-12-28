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
IsFunctionKeyDown(RsKeyCodes keycode)
{
	for (int32 i = 0; i < 12; i++)
	{
		if (i + rsF1 == keycode)
		{
			if (CPad::GetPad(PAD1)->GetF(i))
				return true;
		}
	}

	return false;
}

static bool
IsSpecialKeyDown(RsKeyCodes keycode)
{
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

bool CControllerConfigManager::GetIsKeyboardKeyDown(RsKeyCodes keycode)
{
	if (keycode < 255)
	{
		if (CPad::GetPad(PAD1)->GetChar(keycode))
			return true;
	}

	if (IsFunctionKeyDown(keycode))
		return true;

	return IsSpecialKeyDown(keycode);
}
#endif
