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
IsFunctionKeyJustDown(RsKeyCodes keycode)
{
	for (int32 i = 0; i < 12; i++)
	{
		if (i + rsF1 == keycode)
		{
			if (CPad::GetPad(PAD1)->GetFJustDown(i))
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
	{ rsESC, &CPad::GetEscapeJustDown },
	{ rsINS, &CPad::GetInsertJustDown },
	{ rsDEL, &CPad::GetDeleteJustDown },
	{ rsHOME, &CPad::GetHomeJustDown },
	{ rsEND, &CPad::GetEndJustDown },
	{ rsPGUP, &CPad::GetPageUpJustDown },
	{ rsPGDN, &CPad::GetPageDownJustDown },
	{ rsUP, &CPad::GetUpJustDown },
	{ rsDOWN, &CPad::GetDownJustDown },
	{ rsLEFT, &CPad::GetLeftJustDown },
	{ rsRIGHT, &CPad::GetRightJustDown },
	{ rsSCROLL, &CPad::GetScrollLockJustDown },
	{ rsPAUSE, &CPad::GetPauseJustDown },
	{ rsNUMLOCK, &CPad::GetNumLockJustDown },
	{ rsDIVIDE, &CPad::GetDivideJustDown },
	{ rsTIMES, &CPad::GetTimesJustDown },
	{ rsMINUS, &CPad::GetMinusJustDown },
	{ rsPLUS, &CPad::GetPlusJustDown },
	{ rsPADENTER, &CPad::GetPadEnterJustDown },
	{ rsPADDEL, &CPad::GetPadDelJustDown },
	{ rsPADEND, &CPad::GetPad1JustDown },
	{ rsPADDOWN, &CPad::GetPad2JustDown },
	{ rsPADPGDN, &CPad::GetPad3JustDown },
	{ rsPADLEFT, &CPad::GetPad4JustDown },
	{ rsPAD5, &CPad::GetPad5JustDown },
	{ rsPADRIGHT, &CPad::GetPad6JustDown },
	{ rsPADHOME, &CPad::GetPad7JustDown },
	{ rsPADUP, &CPad::GetPad8JustDown },
	{ rsPADPGUP, &CPad::GetPad9JustDown },
	{ rsPADINS, &CPad::GetPad0JustDown },
	{ rsBACKSP, &CPad::GetBackspaceJustDown },
	{ rsTAB, &CPad::GetTabJustDown },
	{ rsCAPSLK, &CPad::GetCapsLockJustDown },
	{ rsENTER, &CPad::GetReturnJustDown },
	{ rsLSHIFT, &CPad::GetLeftShiftJustDown },
	{ rsSHIFT, &CPad::GetShiftJustDown },
	{ rsRSHIFT, &CPad::GetRightShiftJustDown },
	{ rsLCTRL, &CPad::GetLeftCtrlJustDown },
	{ rsRCTRL, &CPad::GetRightCtrlJustDown },
	{ rsLALT, &CPad::GetLeftAltJustDown },
	{ rsRALT, &CPad::GetRightAltJustDown },
	{ rsLWIN, &CPad::GetLeftWinJustDown },
	{ rsRWIN, &CPad::GetRightWinJustDown },
	{ rsAPPS, &CPad::GetAppsJustDown },
};

static bool
IsSpecialKeyJustDown(RsKeyCodes keycode)
{
	for (const tKeyQuestion &row : aKeyQuestions)
		if (row.key == keycode)
			return (CPad::GetPad(PAD1)->*row.isPressed)();
	return false;
}

bool CControllerConfigManager::GetIsKeyboardKeyJustDown(RsKeyCodes keycode)
{
	if (keycode < 255)
	{
		if (CPad::GetPad(PAD1)->GetCharJustDown(keycode))
			return true;
	}

	if (IsFunctionKeyJustDown(keycode))
		return true;

	return IsSpecialKeyJustDown(keycode);
}
#endif
