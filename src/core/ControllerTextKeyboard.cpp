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
IsKeyACharacter(CControllerConfigManager *self, const e_ControllerAction &action, eControllerType type)
{
	return self->GetControllerKeyAssociatedWithAction(action, type) >= 0
		&& self->GetControllerKeyAssociatedWithAction(action, type) <= 255;
}
#endif

#ifdef GTA_PC_CONTROLS
static wchar *
GetTextOfCharacter(char c, wchar *ActionText)
{
	ActionText[0] = CFont::character_code(c);
	if (ActionText[0] == '\0')
		ActionText[0] = CFont::character_code('#');
	ActionText[1] = '\0';
	return ActionText;
}
#endif

#ifdef GTA_PC_CONTROLS
static wchar *
WriteNumberOfPadKey(int32 number, wchar *NewStringWithNumber)
{
	CMessages::InsertNumberInString(TheText.Get("FEC_NMN"), // "NUM~1~"
		number, -1, -1, -1, -1, -1,
		NewStringWithNumber);
	return NewStringWithNumber;
}

struct tKeyText
{
	int32 key;
	const char *text;
};

static const tKeyText aKeyTexts[] = {
	{ rsINS, "FEC_IRT" }, // "INS"
	{ rsDEL, "FEC_DLL" }, // "DEL"
	{ rsHOME, "FEC_HME" }, // "HOME"
	{ rsEND, "FEC_END" }, // "END"
	{ rsPGUP, "FEC_PGU" }, // "PGUP"
	{ rsPGDN, "FEC_PGD" }, // "PGDN"
	{ rsUP, "FEC_UPA" }, // "UP"
	{ rsDOWN, "FEC_DWA" }, // "DOWN"
	{ rsLEFT, "FEC_LFA" }, // "LEFT"
	{ rsRIGHT, "FEC_RFA" }, // "RIGHT"
	{ rsDIVIDE, "FEC_FWS" }, // "NUM /"
	{ rsTIMES, "FEC_STR" }, // "NUM STAR"
	{ rsPLUS, "FEC_PLS" }, // "NUM +"
	{ rsMINUS, "FEC_MIN" }, // "NUM -"
	{ rsPADDEL, "FEC_DOT" }, // "NUM ."
	{ rsNUMLOCK, "FEC_NLK" }, // "NUMLOCK"
	{ rsPADENTER, "FEC_ETR" }, // "ENT"
	{ rsSCROLL, "FEC_SLK" }, // "SCROLL LOCK"
	{ rsPAUSE, "FEC_PSB" }, // "BREAK"
	{ rsBACKSP, "FEC_BSP" }, // "BSPACE"
	{ rsTAB, "FEC_TAB" }, // "TAB"
	{ rsCAPSLK, "FEC_CLK" }, // "CAPSLOCK"
	{ rsENTER, "FEC_RTN" }, // "RET"
	{ rsLSHIFT, "FEC_LSF" }, // "LSHIFT"
	{ rsRSHIFT, "FEC_RSF" }, // "RSHIFT"
	{ rsLCTRL, "FEC_LCT" }, // "LCTRL"
	{ rsRCTRL, "FEC_RCT" }, // "RCTRL"
	{ rsLALT, "FEC_LAL" }, // "LALT"
	{ rsRALT, "FEC_RAL" }, // "RALT"
	{ rsLWIN, "FEC_LWD" }, // "LWIN"
	{ rsRWIN, "FEC_RWD" }, // "RWIN"
	{ rsAPPS, "FEC_WRC" }, // "WINCLICK"
	{ rsSHIFT, "FEC_SFT" }, // "SHIFT"
};

static wchar *
GetTextOfNamedKey(int32 key)
{
	for (const tKeyText &row : aKeyTexts)
		if (row.key == key)
			return TheText.Get(row.text);

	return NULL;
}

static wchar *
GetTextOfSpecialKey(CControllerConfigManager *self, e_ControllerAction action, eControllerType type, int32 key, wchar *NewStringWithNumber)
{
	switch (key)
	{
		case rsF1:
		case rsF2:
		case rsF3:
		case rsF4:
		case rsF5:
		case rsF6:
		case rsF7:
		case rsF8:
		case rsF9:
		case rsF10:
		case rsF11:
		case rsF12:
		{
			CMessages::InsertNumberInString(TheText.Get("FEC_FNC"), // "F~1~"
				self->GetControllerKeyAssociatedWithAction(action, type) - rsESC,
				-1, -1, -1, -1, -1,
				NewStringWithNumber);
			return NewStringWithNumber;
			break;
		}

		case rsPADEND:
		{
			return WriteNumberOfPadKey(1, NewStringWithNumber);
			break;
		}

		case rsPADDOWN:
		{
			return WriteNumberOfPadKey(2, NewStringWithNumber);
			break;
		}

		case rsPADPGDN:
		{
			return WriteNumberOfPadKey(3, NewStringWithNumber);
			break;
		}

		case rsPADLEFT:
		{
			return WriteNumberOfPadKey(4, NewStringWithNumber);
			break;
		}

		case rsPAD5:
		{
			return WriteNumberOfPadKey(5, NewStringWithNumber);
			break;
		}

		case rsPADRIGHT:
		{
			return WriteNumberOfPadKey(6, NewStringWithNumber);
			break;
		}

		case rsPADHOME:
		{
			return WriteNumberOfPadKey(7, NewStringWithNumber);
			break;
		}

		case rsPADUP:
		{
			return WriteNumberOfPadKey(8, NewStringWithNumber);
			break;
		}

		case rsPADPGUP:
		{
			return WriteNumberOfPadKey(9, NewStringWithNumber);
			break;
		}

		case rsPADINS:
		{
			return WriteNumberOfPadKey(0, NewStringWithNumber);
			break;
		}

		default: return GetTextOfNamedKey(key);
	}

	return NULL;
}
#endif

#ifdef GTA_PC_CONTROLS
wchar *CControllerConfigManager::GetControllerSettingTextKeyBoard(e_ControllerAction action, eControllerType type)
{
	static wchar ActionText[50];
	static wchar NewStringWithNumber[30];

	for (int32 i = 0; i < ARRAY_SIZE(ActionText); i++)
		ActionText[i] = '\0';

	if (GetControllerKeyAssociatedWithAction(action, type) == rsNULL)
		return NULL;

	if (IsKeyACharacter(this, action, type))
	{
		char c = GetControllerKeyAssociatedWithAction(action, type);
		if (c == ' ')
			return TheText.Get("FEC_SPC"); // "SPC"
		else
		{
			return GetTextOfCharacter(c, ActionText);
		}
	}
	else
	{
		return GetTextOfSpecialKey(this, action, type, GetControllerKeyAssociatedWithAction(action, type), NewStringWithNumber);
	}

	return NULL;
}
#endif
