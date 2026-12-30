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

typedef bool (CPad::*KeyFunction)(void);

struct tKeyQuestion
{
	RsKeyCodes key;
	KeyFunction isPressed;
};

static const tKeyQuestion aKeyQuestions[] = {
	{ rsESC, &CPad::GetEscape },
	{ rsINS, &CPad::GetInsert },
	{ rsDEL, &CPad::GetDelete },
	{ rsHOME, &CPad::GetHome },
	{ rsEND, &CPad::GetEnd },
	{ rsPGUP, &CPad::GetPageUp },
	{ rsPGDN, &CPad::GetPageDown },
	{ rsUP, &CPad::GetUp },
	{ rsDOWN, &CPad::GetDown },
	{ rsLEFT, &CPad::GetLeft },
	{ rsRIGHT, &CPad::GetRight },
	{ rsSCROLL, &CPad::GetScrollLock },
	{ rsPAUSE, &CPad::GetPause },
	{ rsNUMLOCK, &CPad::GetNumLock },
	{ rsDIVIDE, &CPad::GetDivide },
	{ rsTIMES, &CPad::GetTimes },
	{ rsMINUS, &CPad::GetMinus },
	{ rsPLUS, &CPad::GetPlus },
	{ rsPADENTER, &CPad::GetPadEnter },
	{ rsPADDEL, &CPad::GetPadDel },
	{ rsPADEND, &CPad::GetPad1 },
	{ rsPADDOWN, &CPad::GetPad2 },
	{ rsPADPGDN, &CPad::GetPad3 },
	{ rsPADLEFT, &CPad::GetPad4 },
	{ rsPAD5, &CPad::GetPad5 },
	{ rsPADRIGHT, &CPad::GetPad6 },
	{ rsPADHOME, &CPad::GetPad7 },
	{ rsPADUP, &CPad::GetPad8 },
	{ rsPADPGUP, &CPad::GetPad9 },
	{ rsPADINS, &CPad::GetPad0 },
	{ rsBACKSP, &CPad::GetBackspace },
	{ rsTAB, &CPad::GetTab },
	{ rsCAPSLK, &CPad::GetCapsLock },
	{ rsENTER, &CPad::GetEnter },
	{ rsLSHIFT, &CPad::GetLeftShift },
	{ rsSHIFT, &CPad::GetShift },
	{ rsRSHIFT, &CPad::GetRightShift },
	{ rsLCTRL, &CPad::GetLeftCtrl },
	{ rsRCTRL, &CPad::GetRightCtrl },
	{ rsLALT, &CPad::GetLeftAlt },
	{ rsRALT, &CPad::GetRightAlt },
	{ rsLWIN, &CPad::GetLeftWin },
	{ rsRWIN, &CPad::GetRightWin },
	{ rsAPPS, &CPad::GetApps },
};

static bool
IsSpecialKeyDown(RsKeyCodes keycode)
{
	for (const tKeyQuestion &row : aKeyQuestions)
		if (row.key == keycode)
			return (CPad::GetPad(PAD1)->*row.isPressed)();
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
